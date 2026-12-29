# Raspberry Pi action candidates: interfaces

Static source scan, 2026-12-24. Rows group authored requests by source, control, event, request kind and parameter names. Counts include repeated responsive variants. Source links and hashes identify the scanned snapshot; inspect the source for exact parameter values and conditions.

Guard variants count distinct literal ancestor `when`, `visible_when`, `enabled_when` and visible/enabled bindings, including empty sets. The scan does not resolve navigation, runtime values, generated or dynamic actions, package membership, plugin effects, host authorization, feedback or controller compatibility. A row is not a support claim.



## cnc

### [examples/interface-sets/cnc/coordinate-g59-1.yaml](../../examples/interface-sets/cnc/coordinate-g59-1.yaml)

Source SHA-256: `741c3f485060c1e899b9cb53e3314c0ee75268f49cf4fd555a27ee8cbbb2d086`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/cnc/coordinate-g59-2.yaml](../../examples/interface-sets/cnc/coordinate-g59-2.yaml)

Source SHA-256: `267431525f8204d974e7b95160f643f6083af7a63e2deb77d3133ad6edae31c0`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/cnc/coordinate-g59-3.yaml](../../examples/interface-sets/cnc/coordinate-g59-3.yaml)

Source SHA-256: `dba70f51d7bce1c09ce3a8df045926671779b711971f31cd43a08fabbb7a7c33`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/cnc/fans.yaml](../../examples/interface-sets/cnc/fans.yaml)

Source SHA-256: `7aeac2d091de44e629b9971dfa485fa78fa81c48a4dc11a49bb83e628e30eacd`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| fan_off; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| fan_switch; switch | change | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |

### [examples/interface-sets/cnc/file-actions.yaml](../../examples/interface-sets/cnc/file-actions.yaml)

Source SHA-256: `bd464d5a759fb1fb6e6fa230d135e55dc6728ed87e1dd6c6b5da64ea37c09c04`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| confirm_delete; button; Confirm delete | activate | job_delete (intent.path) | 1 | 1 | 7 |
| confirm_move; button; Confirm move | activate | job_move (intent.path, intent.target) | 1 | 1 | 7 |

### [examples/interface-sets/cnc/job-review.yaml](../../examples/interface-sets/cnc/job-review.yaml)

Source SHA-256: `a1fc1866e8435e36ba1f8d9162a5f1fc954b134f05c13b3a37fbb5895106e9c4`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n21; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n22; button; Refresh | activate | refresh_status | 1 | 1 | 5 |
| n24; button; Refresh | activate | refresh_status | 1 | 1 | 2 |
| review-start; button; Start | activate | job_start (intent.path) | 1 | 1 | 8 |

### [examples/interface-sets/cnc/job.yaml](../../examples/interface-sets/cnc/job.yaml)

Source SHA-256: `ffeba8cf48ccf01bb347a102c9fc519d9b2756ce082b0978c4ca77d37f3d1e9d`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n30; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n31; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n49; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n50; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n57; button; Resume | activate | job_resume | 1 | 1 | 1 |
| n58; button; Resume | activate | job_resume | 1 | 1 | 6 |
| operator_pause; button; Pause | activate | job_pause | 1 | 1 | 7 |

### [examples/interface-sets/cnc/run-cnc.yaml](../../examples/interface-sets/cnc/run-cnc.yaml)

Source SHA-256: `b0dc404a856f29d9ff2b9fc7aabf12985cd253edab59c597c70a2377aafcb723`.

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

### [examples/interface-sets/cnc/switches.yaml](../../examples/interface-sets/cnc/switches.yaml)

Source SHA-256: `c6e5f5a649925e95cbacbdd779c199a75150a367ae094c69665f3a1df637c77a`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| switch_off; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| switch_switch; switch | change | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |

### [examples/interface-sets/cnc/zero-g59-1.yaml](../../examples/interface-sets/cnc/zero-g59-1.yaml)

Source SHA-256: `380b513e18237762ca3e772d7dba02a69b24c0eff12db9ba773cf04f3f333d8c`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.1 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.1 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.1 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.1 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.1 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.1 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

### [examples/interface-sets/cnc/zero-g59-2.yaml](../../examples/interface-sets/cnc/zero-g59-2.yaml)

Source SHA-256: `a4520be0b8856b9869256e1d0f9ddf2f286225d506fa15e778f7d51d5dac2c9d`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.2 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.2 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.2 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.2 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.2 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.2 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

### [examples/interface-sets/cnc/zero-g59-3.yaml](../../examples/interface-sets/cnc/zero-g59-3.yaml)

Source SHA-256: `dc7e7a33941ca23b1c96f47c3d6f8db84d764f28206547d793d5578620624cdb`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.3 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.3 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.3 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.3 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.3 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.3 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |


## printer

### [examples/interface-sets/printer/coordinate-g59-1.yaml](../../examples/interface-sets/printer/coordinate-g59-1.yaml)

Source SHA-256: `87bbf5e17ac76d1c831b1181bf9a1ebfea31539b756a20c67ee9db76789cb5c0`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/printer/coordinate-g59-2.yaml](../../examples/interface-sets/printer/coordinate-g59-2.yaml)

Source SHA-256: `6ae72d6be7bd0931b6d2527ea8307ab999dbf644ab04433ad7961f7db9c281a7`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/printer/coordinate-g59-3.yaml](../../examples/interface-sets/printer/coordinate-g59-3.yaml)

Source SHA-256: `da02faa30fe0a2e3e038483ef2d7d9c53f8be88e6efb47b747265ee696e1a72a`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/printer/fans.yaml](../../examples/interface-sets/printer/fans.yaml)

Source SHA-256: `9e74c9de3e7623023ac8719e8f7a52c954dd05de14d0f4b6fd14066c0dfb9912`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| fan_off; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| fan_switch; switch | change | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |

### [examples/interface-sets/printer/file-actions.yaml](../../examples/interface-sets/printer/file-actions.yaml)

Source SHA-256: `51857d5324a3ca3b5d64a14804610c7088ad0c53fe8276b486751f34c2b96b41`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| confirm_delete; button; Confirm delete | activate | job_delete (intent.path) | 1 | 1 | 7 |
| confirm_move; button; Confirm move | activate | job_move (intent.path, intent.target) | 1 | 1 | 7 |

### [examples/interface-sets/printer/job-review.yaml](../../examples/interface-sets/printer/job-review.yaml)

Source SHA-256: `63388a763449524b703c05b54006f4f934e606f5da932327ac34a1eea0ef30c7`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n19; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n20; button; Refresh | activate | refresh_status | 1 | 1 | 5 |
| n22; button; Refresh | activate | refresh_status | 1 | 1 | 2 |
| review-start; button; Start | activate | job_start (intent.path) | 1 | 1 | 8 |

### [examples/interface-sets/printer/job.yaml](../../examples/interface-sets/printer/job.yaml)

Source SHA-256: `fdb86610af868729a62f41bde5c34bcfdb9825d39aa9a036e8d06db4bd00e1af`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n30; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n31; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n49; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n50; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n57; button; Resume | activate | job_resume | 1 | 1 | 1 |
| n58; button; Resume | activate | job_resume | 1 | 1 | 6 |
| operator_pause; button; Pause | activate | job_pause | 1 | 1 | 7 |

### [examples/interface-sets/printer/run-printer.yaml](../../examples/interface-sets/printer/run-printer.yaml)

Source SHA-256: `7f91f2dbc3617c53fe3034b619e839003729e89fdfaa7e2324be720ab4039cf5`.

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

### [examples/interface-sets/printer/switches.yaml](../../examples/interface-sets/printer/switches.yaml)

Source SHA-256: `9477fa2e89e7d9de532e76ba90ad183d8704dae86231217a73dc3d88e422461b`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| switch_off; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| switch_switch; switch | change | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |

### [examples/interface-sets/printer/zero-g59-1.yaml](../../examples/interface-sets/printer/zero-g59-1.yaml)

Source SHA-256: `e93b352dd6fbec90185d2d1b39dbeffb1666732337619a12707a552be034675e`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.1 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.1 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.1 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.1 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.1 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.1 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

### [examples/interface-sets/printer/zero-g59-2.yaml](../../examples/interface-sets/printer/zero-g59-2.yaml)

Source SHA-256: `9375a15845052d778b2e926341337f9ca749328227ee14dc6dd3d4fef92becd1`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.2 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.2 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.2 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.2 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.2 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.2 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

### [examples/interface-sets/printer/zero-g59-3.yaml](../../examples/interface-sets/printer/zero-g59-3.yaml)

Source SHA-256: `4d818a6320f07799c1c905c874aca2b3382662e5cba7171e33f080e550e98c97`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.3 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.3 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.3 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.3 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.3 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.3 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |


## laser

### [examples/interface-sets/laser/coordinate-g59-1.yaml](../../examples/interface-sets/laser/coordinate-g59-1.yaml)

Source SHA-256: `532fdf971674dd33c75cb80296bfc94d947bf0460bb75bb3ec7ddaa7ec4b6f9f`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/laser/coordinate-g59-2.yaml](../../examples/interface-sets/laser/coordinate-g59-2.yaml)

Source SHA-256: `a6150508c27dd9a15cf13484ef7fe30621f93b2f17ebd119eab32f9a5b36fe3d`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/laser/coordinate-g59-3.yaml](../../examples/interface-sets/laser/coordinate-g59-3.yaml)

Source SHA-256: `ae897e5b4d892be0a1a6ab38131b01b2c1a95b7340d6510f9e7c17a239558bb0`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n7; button; Select G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n8; button; Select G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |

### [examples/interface-sets/laser/fans.yaml](../../examples/interface-sets/laser/fans.yaml)

Source SHA-256: `e842fa46f71d4ad36e4fb3eaed022f55424c180240b84b3e00723511087db48a`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| fan_off; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| fan_switch; switch | change | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |

### [examples/interface-sets/laser/file-actions.yaml](../../examples/interface-sets/laser/file-actions.yaml)

Source SHA-256: `0b2240f8921fabab0a2828a9d2fe61883ccee475a916f6390ba652eddb41a5c1`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| confirm_delete; button; Confirm delete | activate | job_delete (intent.path) | 1 | 1 | 7 |
| confirm_move; button; Confirm move | activate | job_move (intent.path, intent.target) | 1 | 1 | 7 |

### [examples/interface-sets/laser/job-review.yaml](../../examples/interface-sets/laser/job-review.yaml)

Source SHA-256: `b7c23dca1e380fd3cbcfec09513a3ca25220794e9b8fb8991b54158664fb4d9b`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n21; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n22; button; Refresh | activate | refresh_status | 1 | 1 | 5 |
| n24; button; Refresh | activate | refresh_status | 1 | 1 | 2 |
| review-start; button; Start | activate | job_start (intent.path) | 1 | 1 | 8 |

### [examples/interface-sets/laser/job.yaml](../../examples/interface-sets/laser/job.yaml)

Source SHA-256: `d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n30; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n31; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n49; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n50; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n57; button; Resume | activate | job_resume | 1 | 1 | 1 |
| n58; button; Resume | activate | job_resume | 1 | 1 | 6 |
| operator_pause; button; Pause | activate | job_pause | 1 | 1 | 7 |

### [examples/interface-sets/laser/override-adjust.yaml](../../examples/interface-sets/laser/override-adjust.yaml)

Source SHA-256: `ace73051b301413ac2fb77dbfe33fbb568fba8f6405770708bcdeab5ff0d895c`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n25; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n26; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n27; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |

### [examples/interface-sets/laser/override-overview.yaml](../../examples/interface-sets/laser/override-overview.yaml)

Source SHA-256: `a98fc89e409beee201f3ac1dc77fbfd2891b2b024c9bf3f5d0ed93fd5a04c896`.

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

### [examples/interface-sets/laser/run-laser.yaml](../../examples/interface-sets/laser/run-laser.yaml)

Source SHA-256: `fe65a0b7e2410756588d69a3a2a1d233b170d9bbfde876f548221402fe02e65b`.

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

### [examples/interface-sets/laser/switches.yaml](../../examples/interface-sets/laser/switches.yaml)

Source SHA-256: `69fb0a43e513ad8b95afe3a5f1a3439c906293b241bc3e78fe4808c54764611f`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| switch_off; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| switch_switch; switch | change | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |

### [examples/interface-sets/laser/zero-g59-1.yaml](../../examples/interface-sets/laser/zero-g59-1.yaml)

Source SHA-256: `a898e2e34f2c65e54c04021426cdfcd56c87a3f8fdb0290581eda83ea6e66bea`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.1 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.1 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.1 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.1 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.1 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.1 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

### [examples/interface-sets/laser/zero-g59-2.yaml](../../examples/interface-sets/laser/zero-g59-2.yaml)

Source SHA-256: `9b5a2dc133e5b1f6d275c753f6e1052cf002a7a549b075c17e91c694799ad7d5`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.2 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.2 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.2 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.2 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.2 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.2 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

### [examples/interface-sets/laser/zero-g59-3.yaml](../../examples/interface-sets/laser/zero-g59-3.yaml)

Source SHA-256: `d2e9caef6b1c9e916e121bc1515246641f81ebfb8840361e66a7b3e2cfefa699`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G59.3 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n10; button; Zero G59.3 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.3 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G59.3 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n12; button; Zero G59.3 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 6 |
| n9; button; Zero G59.3 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |

