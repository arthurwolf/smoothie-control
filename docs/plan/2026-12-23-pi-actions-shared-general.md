# Raspberry Pi action candidates: shared-general

Static source scan, 2026-12-24. Rows group authored requests by source, control, event, request kind and parameter names. Counts include repeated responsive variants. Source links and hashes identify the scanned snapshot; inspect the source for exact parameter values and conditions.

Guard variants count distinct literal ancestor `when`, `visible_when`, `enabled_when` and visible/enabled bindings, including empty sets. The scan does not resolve navigation, runtime values, generated or dynamic actions, package membership, plugin effects, host authorization, feedback or controller compatibility. A row is not a support claim.



## shared-common

### [examples/shared-screens/machine-v1/common/absolute-move.yaml](../../examples/shared-screens/machine-v1/common/absolute-move.yaml)

Source SHA-256: `8d1272c3e83e27bf219ccbdbe80c211d2802a381530c5d4d8d1b3237d789f1dc`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| absolute_work_area; canvas | activate | move_absolute_xy (if, intent.absolute_target, intent.feed_rate) | 1 | 1 | 4 |
| n17; button; Go | activate | move_absolute_xy (if, intent.absolute_target, intent.feed_rate) | 1 | 1 | 1 |
| n19; button; Go | activate | move_absolute_xy (if, intent.absolute_target, intent.feed_rate) | 1 | 1 | 2 |
| n20; button; Go | activate | move_absolute_xy (if, intent.absolute_target, intent.feed_rate) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/common/babystep.yaml](../../examples/shared-screens/machine-v1/common/babystep.yaml)

Source SHA-256: `e2e75910e287d21ccf1bb6d793df41ee517230ebc14e9109485f5191dde4e6d9`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Z 0.01 mm | activate | set_babystep (intent.axis, intent.delta) | 2 | 1 | 7 |
| n11; button; Z 0.01 mm | activate | set_babystep (intent.axis, intent.delta) | 1 | 1 | 6 |
| n9; button; Z 0.01 mm | activate | set_babystep (intent.axis, intent.delta) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/common/cancel-confirm.yaml](../../examples/shared-screens/machine-v1/common/cancel-confirm.yaml)

Source SHA-256: `679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Cancel job now | activate | job_cancel (intent.path) | 1 | 1 | 6 |
| n10; button; Cancel | activate | job_cancel (intent.path) | 1 | 1 | 1 |
| n9; button; Cancel job now | activate | job_cancel (intent.path) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/common/connection-alt.yaml](../../examples/shared-screens/machine-v1/common/connection-alt.yaml)

Source SHA-256: `6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n13; button; Check controller firmware | activate | query (intent.query_kind) | 1 | 1 | 1 |
| n14; button; Check controller firmware | activate | query (intent.query_kind) | 1 | 1 | 9 |
| n8; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n9; button; Refresh | activate | refresh_status | 1 | 1 | 9 |

### [examples/shared-screens/machine-v1/common/connection.yaml](../../examples/shared-screens/machine-v1/common/connection.yaml)

Source SHA-256: `b3ac47fea753d78acc7f1debd194beed18c288413bf3959628a293b2e7f3f9d9`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n13; button; Check controller firmware | activate | query (intent.query_kind) | 1 | 1 | 1 |
| n14; button; Check controller firmware | activate | query (intent.query_kind) | 1 | 1 | 9 |
| n8; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n9; button; Refresh | activate | refresh_status | 1 | 1 | 9 |

### [examples/shared-screens/machine-v1/common/filament.yaml](../../examples/shared-screens/machine-v1/common/filament.yaml)

Source SHA-256: `9c7773894fd9995bfef4fb41b8ef89c9186b62ae549284bc79126710002b7da3`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| filament_load_1; button; Load 1 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 7 |
| filament_load_5; button; Load 5 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 7 |
| filament_unload_1; button; Unload 1 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 7 |
| filament_unload_5; button; Unload 5 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 7 |
| n13; button; Check controller firmware | activate | query (intent.query_kind) | 1 | 1 | 1 |
| n14; button; Check controller firmware | activate | query (intent.query_kind) | 1 | 1 | 6 |

### [examples/shared-screens/machine-v1/common/homing.yaml](../../examples/shared-screens/machine-v1/common/homing.yaml)

Source SHA-256: `0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n11; button; Reference Y | activate | home (intent.axes) | 1 | 1 | 6 |
| n12; button; Reference Y | activate | home (intent.axes) | 1 | 1 | 2 |
| n14; button; Reference Z | activate | home (intent.axes) | 1 | 1 | 6 |
| n15; button; Reference Z | activate | home (intent.axes) | 1 | 1 | 2 |
| n17; button; Reference A | activate | home (intent.axes) | 1 | 1 | 6 |
| n18; button; Reference A | activate | home (intent.axes) | 1 | 1 | 2 |
| n20; button; Reference B | activate | home (intent.axes) | 1 | 1 | 6 |
| n21; button; Reference B | activate | home (intent.axes) | 1 | 1 | 2 |
| n23; button; Reference C | activate | home (intent.axes) | 1 | 1 | 6 |
| n24; button; Reference C | activate | home (intent.axes) | 1 | 1 | 2 |
| n28; button; Refresh | activate | query (intent.query_kind) | 1 | 1 | 6 |
| n29; button; Refresh | activate | query (intent.query_kind) | 1 | 1 | 2 |
| n8; button; Reference X | activate | home (intent.axes) | 1 | 1 | 6 |
| n9; button; Reference X | activate | home (intent.axes) | 1 | 1 | 2 |

### [examples/shared-screens/machine-v1/common/job-review.yaml](../../examples/shared-screens/machine-v1/common/job-review.yaml)

Source SHA-256: `0b1bc228d7bcc25c1738bbe0a6aaebfe01c665ffae53ed6e4e1ca6b8244a8572`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n19; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n20; button; Refresh | activate | refresh_status | 1 | 1 | 5 |
| n22; button; Refresh | activate | refresh_status | 1 | 1 | 2 |
| review-start; button; Start | activate | job_start (intent.path) | 1 | 1 | 8 |

### [examples/shared-screens/machine-v1/common/job.yaml](../../examples/shared-screens/machine-v1/common/job.yaml)

Source SHA-256: `23800ad4029c624f336bd886c2f2a821133c766ae8d04023622f665cb45cc682`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n30; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n31; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n49; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n50; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n57; button; Resume | activate | job_resume | 1 | 1 | 1 |
| n58; button; Resume | activate | job_resume | 1 | 1 | 6 |
| operator_pause; button; Pause | activate | job_pause | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/common/probe.yaml](../../examples/shared-screens/machine-v1/common/probe.yaml)

Source SHA-256: `76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n9; button; Refresh | activate | refresh_status | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/common/spindle-alt.yaml](../../examples/shared-screens/machine-v1/common/spindle-alt.yaml)

Source SHA-256: `dada4c19feb99368905f25cf75ae9a3dc4afcb6807b6cba9c4191b7b660b44af`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n14; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n15; button; 500 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n15; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n16; button; 1000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n16; button; 500 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n17; button; 1000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n17; button; 3000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n18; button; 3000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n18; button; 6000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n19; button; 6000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n20; button; Off · 0% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n21; button; 10% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n21; button; Off · 0% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n22; button; 10% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n22; button; 25% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n23; button; 25% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n23; button; 50% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n24; button; 50% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n24; button; 75% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n25; button; 100% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n25; button; 75% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n26; button; 100% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/common/spindle.yaml](../../examples/shared-screens/machine-v1/common/spindle.yaml)

Source SHA-256: `9e8a432a00d3c8e41e70d5f32ec27e8291e6c76618e42f517ff79526b2e6ad82`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n14; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n15; button; 500 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n15; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n16; button; 1000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n16; button; 500 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n17; button; 1000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n17; button; 3000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n18; button; 3000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n18; button; 6000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n19; button; 6000 rpm | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n20; button; Off · 0% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n21; button; 10% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n21; button; Off · 0% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n22; button; 10% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n22; button; 25% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n23; button; 25% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n23; button; 50% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n24; button; 50% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n24; button; 75% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n25; button; 100% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n25; button; 75% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |
| n26; button; 100% | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/common/status.yaml](../../examples/shared-screens/machine-v1/common/status.yaml)

Source SHA-256: `a74d8c1f80e286712f282b6e91589e8adcf72a2256959cc9cbfd4bd9fe98cdb1`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n8; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n9; button; Refresh | activate | refresh_status | 1 | 1 | 6 |

### [examples/shared-screens/machine-v1/common/stop.yaml](../../examples/shared-screens/machine-v1/common/stop.yaml)

Source SHA-256: `b5064a61917b5fc66b61c7d75cbbd4e24e34d44f0966b86b2b1969f86592bcf1`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| operator_stop; button; Stop | activate | stop | 1 | 1 | 8 |

### [examples/shared-screens/machine-v1/common/z-offset-alt.yaml](../../examples/shared-screens/machine-v1/common/z-offset-alt.yaml)

Source SHA-256: `08cdc350aece726fce842b76a236c5cb7052c8b82146795f585e846f9a7f0dbe`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n12; button; Apply home Z offset | activate | set_z_offset (intent.value) | 1 | 1 | 2 |
| n8; button; Apply home Z offset | activate | set_z_offset (intent.value) | 1 | 1 | 1 |
| n9; button; Apply home Z offset | activate | set_z_offset (intent.value) | 1 | 1 | 5 |

### [examples/shared-screens/machine-v1/common/z-offset.yaml](../../examples/shared-screens/machine-v1/common/z-offset.yaml)

Source SHA-256: `374e268c0b5469be22ced58d8388404d627a243a2371b4428bc005fa391cfe83`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n12; button; Apply home Z offset | activate | set_z_offset (intent.value) | 1 | 1 | 2 |
| n8; button; Apply home Z offset | activate | set_z_offset (intent.value) | 1 | 1 | 1 |
| n9; button; Apply home Z offset | activate | set_z_offset (intent.value) | 1 | 1 | 5 |

### [examples/shared-screens/machine-v1/common/zero-confirm.yaml](../../examples/shared-screens/machine-v1/common/zero-confirm.yaml)

Source SHA-256: `0cfe4f4c5d0bfc331795ae63134feeb791d4bb84555da4c2bf8057f6352e74ea`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G54 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n10; button; Zero G54 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 7 |
| n11; button; Zero G54 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 7 |
| n8; button; Zero G54 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n9; button; Zero G54 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 7 |
| n9; button; Zero G54 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |


## shared-connection

### [examples/shared-screens/machine-v1/connection/console.yaml](../../examples/shared-screens/machine-v1/connection/console.yaml)

Source SHA-256: `5ca2037dd88eb7289ea67c0daa32145ad13aee005203fde42227bdd275b481b0`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Send command | activate | console_command (intent.text) | 1 | 1 | 1 |
| n8; button; Send command | activate | console_command (intent.text) | 1 | 1 | 6 |

### [examples/shared-screens/machine-v1/connection/discovery.yaml](../../examples/shared-screens/machine-v1/connection/discovery.yaml)

Source SHA-256: `25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n6; button; Read machine configuration | activate | query (intent.query_kind) | 1 | 1 | 1 |
| n7; button; Read machine configuration | activate | query (intent.query_kind) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/connection/review.yaml](../../examples/shared-screens/machine-v1/connection/review.yaml)

Source SHA-256: `720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Refresh | activate | refresh_status | 1 | 1 | 9 |
| n9; button; Refresh | activate | refresh_status | 1 | 1 | 1 |


## shared-diagnostics

### [examples/shared-screens/machine-v1/diagnostics/alarms.yaml](../../examples/shared-screens/machine-v1/diagnostics/alarms.yaml)

Source SHA-256: `9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n18; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n19; button; Refresh | activate | refresh_status | 1 | 1 | 6 |

### [examples/shared-screens/machine-v1/diagnostics/overview.yaml](../../examples/shared-screens/machine-v1/diagnostics/overview.yaml)

Source SHA-256: `601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n8; button; Refresh | activate | refresh_status | 1 | 1 | 7 |


## shared-information

### [examples/shared-screens/machine-v1/information/live-inputs.yaml](../../examples/shared-screens/machine-v1/information/live-inputs.yaml)

Source SHA-256: `3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n5; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n6; button; Refresh | activate | refresh_status | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/information/live-job-time.yaml](../../examples/shared-screens/machine-v1/information/live-job-time.yaml)

Source SHA-256: `f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n19; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n20; button; Refresh | activate | refresh_status | 1 | 1 | 6 |

### [examples/shared-screens/machine-v1/information/live-power.yaml](../../examples/shared-screens/machine-v1/information/live-power.yaml)

Source SHA-256: `06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n5; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n6; button; Refresh | activate | refresh_status | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/information/observe-axis.yaml](../../examples/shared-screens/machine-v1/information/observe-axis.yaml)

Source SHA-256: `2d41a275046da9f901e4189f7fc780fb2efe007cc8507ec20a19fe07edd881c5`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n8; button; Refresh | activate | refresh_status | 1 | 1 | 5 |
| screen action | on_enter | query (if, intent.query_kind) | 1 | 1 | 1 |


## shared-jobs

### [examples/shared-screens/machine-v1/jobs/controller-files.yaml](../../examples/shared-screens/machine-v1/jobs/controller-files.yaml)

Source SHA-256: `03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| controller_files; list | change | job_list (if, intent.path) | 1 | 2 | 7 |
| controller_files; list | submit | job_list (if, intent.path) | 1 | 2 | 7 |
| file_choose; button; Select file | activate | job_select (intent.path) | 1 | 1 | 2 |
| file_choose; button; Select | activate | job_select (intent.path) | 1 | 1 | 5 |
| file_search; button; Find in folder | activate | job_list (intent.path, intent.prefix) | 1 | 2 | 7 |
| n23; button; Select entered path | activate | job_select (intent.path) | 1 | 1 | 1 |
| n24; button; Select entered path | activate | job_select (intent.path) | 1 | 2 | 6 |
| n7; button; Reload | activate | job_list (intent.path) | 1 | 1 | 1 |
| n8; button; Refresh | activate | job_list (intent.path) | 1 | 1 | 2 |
| n8; button; Reload | activate | job_list (intent.path) | 1 | 1 | 4 |
| screen action | on_enter | job_list (if, intent.path) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/jobs/file-browser.yaml](../../examples/shared-screens/machine-v1/jobs/file-browser.yaml)

Source SHA-256: `311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| controller_files; list | change | job_list (if, intent.path) | 1 | 2 | 7 |
| controller_files; list | submit | job_list (if, intent.path) | 1 | 2 | 7 |
| file_choose; button; Select file | activate | job_select (intent.path) | 1 | 1 | 2 |
| file_choose; button; Select | activate | job_select (intent.path) | 1 | 1 | 5 |
| file_search; button; Find in folder | activate | job_list (intent.path, intent.prefix) | 1 | 2 | 7 |
| n23; button; Select entered path | activate | job_select (intent.path) | 1 | 1 | 1 |
| n24; button; Select entered path | activate | job_select (intent.path) | 1 | 2 | 6 |
| n7; button; Reload | activate | job_list (intent.path) | 1 | 1 | 1 |
| n8; button; Refresh | activate | job_list (intent.path) | 1 | 1 | 2 |
| n8; button; Reload | activate | job_list (intent.path) | 1 | 1 | 4 |
| screen action | on_enter | job_list (if, intent.path) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/jobs/recovery.yaml](../../examples/shared-screens/machine-v1/jobs/recovery.yaml)

Source SHA-256: `1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Refresh | activate | refresh_status | 1 | 1 | 7 |
| n9; button; Refresh | activate | refresh_status | 1 | 1 | 1 |

